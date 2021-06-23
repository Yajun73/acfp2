<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<link href="./assets/toastr.min.css" rel="stylesheet">
	<title>Webview-Register Map</title>
	<style>

	</style>
</head>

<?php
	$page_size = 4*1024; //4k

	function get_td_style ()
	{
		echo "#DDDDFF";
	}
?>
<body>

	<?php include 'menu.php' ?>

	<div class="row">
		<h3>
			Flash View - S25FL064

			&nbsp;&nbsp;
			<select id="pages" onChange="switch_page()">
			<?php

				if(isset($_GET['page'])) {
					// page index exists
					$select_addr 	= (int)$_GET['page'];
				}
				else
					$select_addr 	= 65536; //0x10000

				$reg_start 	= 65536; //0x10000
				$reg_end 	= $reg_start + 2*1024*1024; //0x210000
				for($i=$reg_start; $i<=$reg_end; $i=$i+$page_size) {
			?>
				<option <?= ($i==$select_addr)?"selected":"" ?> value="<?= $i ?>"><?= "0x".dechex($i) ?></option>
			<?php } ?>
			</select>


			<span class="pull-right">
				<span id="loading"><img src="assets/imgs/upload.gif" width="24"></span>
				<!-- <a style="cursor: hand" onclick="checksum_all_and_tag1()">Checksum</a>
				&nbsp;&nbsp;&nbsp;&nbsp;

				<a style="cursor: hand" data-toggle="modal" data-target="#myModal1">Data Check</a>
				&nbsp;&nbsp;&nbsp;&nbsp;
				<a style="cursor: hand" onclick="get_part()" >Update 8000~81FF</a> -->
				&nbsp;&nbsp;&nbsp;&nbsp;
				<a style="cursor: hand" onclick="get_all()">Update All</a>
			</span>
		</h3>

		<div class="col-md-12">
			<table id="t_reg_map" class="table table-hover table-condensed"> 
				<tr>
					<th></th>
					<th>0x0</th>
					<th>0x1</th>
					<th>0x2</th>
					<th>0x3</th>
					<th>0x4</th>
					<th>0x5</th>
					<th>0x6</th>
					<th>0x7</th>
					<th>0x8</th>
					<th>0x9</th>
					<th>0xA</th>
					<th>0xB</th>
					<th>0xC</th>
					<th>0xD</th>
					<th>0xE</th>
					<th>0xF</th>
				</tr>
			<?php 
				if(isset($_GET['page'])) {
					// page index exists
					$reg_start 	= (int)$_GET['page'];
				}
				else
					$reg_start 	= 65536; //0x10000

				$reg_end 	= $reg_start + $page_size; //
				for($i=$reg_start; $i<=$reg_end; $i=$i+16) 
				// for($i=$reg_start; 
				// 	($i>=$reg_start && $i<36608) || ($i>36863 && $i<40960) || ($i>45055 && $i<=$reg_end); 
				// 	$i=$i+16) 
				{
			?>	
			<tr>
				<th width="10%">
					<a name="<?= strtoupper(dechex($i)) ?>" style="cursor:hand" onclick="getRegVal(<?= $i ?>)">
					<?= '0x' . strtoupper(dechex($i)) ?> 
					</a>
					<a href="#top" title="go to top"><i class="glyphicon glyphicon-menu-up pull-right"></i></a>
				</th>

				<?php 
					for($j=0; $j<16; $j++) 
					{ 
						$reg_cell = $i + $j;
				?>
				<td id="cell_<?= $i ?>_<?= $j ?>" class="<?= '0x' . strtoupper(dechex($reg_cell)) ?>" title="<?= '0x' . strtoupper(dechex($reg_cell)) ?>" style="background: <?php get_td_style() ?>">
					0
				</td>
				<?php } ?>
			</tr>
		<?php } ?>
			</table>

		</div>

	</div>

	<br><br>


	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script src="./assets/toastr.min.js"></script>	

	<script type="text/javascript">
		$("#loading").hide();

		function sleep (time) {
			return new Promise((resolve) => setTimeout(resolve, time));
		}

		toastr.options = {
			  "closeButton": false,
			  "debug": false,
			  "newestOnTop": false,
			  "progressBar": false,
			  "positionClass": "toast-top-center",
			  "preventDuplicates": false,
			  "onclick": null,
			  "showDuration": "100000", //100s
			  "hideDuration": "100000", //100s
			  "timeOut": "100000", //100s
			  "extendedTimeOut": "1000",
			  "showEasing": "swing",
			  "hideEasing": "linear",
			  "showMethod": "fadeIn",
			  "hideMethod": "fadeOut"
			};

		function getRegVal(reg)
		{
			//alert("get: " + reg);
			url = "cgi/cgi_reg.php?opt=get_flash&reg=" + reg;
			$.get(url, function(data, status){
				//d = JSON.parse(data);
				//console.log(data);
				d = data.split(',');
				//console.log(d);
				for(i=0; i<16; i++)
				{
					reg_val = "0x" + (parseInt(d[i]).toString(16)).toUpperCase();
					cell_info = "<span style='font-weight:bolder;'> " + reg_val + "</span>";

					$("#cell_" + reg + "_" + i).html(cell_info);
				}
			
			});
		}

		function get_all()
		{
			page_size=<?= (int)$page_size ?>;
			//$("#loading").show();

			toastr["warning"]("updating, please wait ...");
			
			addr = parseInt($("#pages option:selected").val());
			console.log(addr);
			console.log(page_size);

			for(reg=addr; reg<=addr+page_size; reg=reg+16 )
			{
				getRegVal(reg);
			}

			sleep(100*1000).then(() => {
			   toastr["success"]("update completed!");
			})
			//$("#loading").hide();						
		}

		function switch_page() {
			addr = $("#pages option:selected").val();
			console.log(addr);
			location.href="flash.php?page=" + addr;
		}

		$(document).ready(function(){


			
		});
	</script>

</body>
</html>
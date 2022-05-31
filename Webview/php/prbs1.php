<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<title>PRBS</title>
	<style>
		.panel-body {
		padding: 15px;
		padding-bottom: 0px;
		}
	</style>
</head>

<body>

	<?php include 'menu.php' ?>

	<div class="alert alert-info alert-dismissible" role="alert" id="info_bar">
	  <button type="button" class="close" data-dismiss="alert" aria-label="Close">
	  	<span aria-hidden="true">&times;</span>
	  </button>
	  <i class="fa fa-exclamation-triangle"></i>&nbsp;
	  <span id="info_bar_text"> connect info </span>
	</div>

	<!-- 	<h1>Settings</h1> -->
	<div class="row">

	<div class="col-md-6">
		      <div class="panel panel-default">
              <div class="panel-heading">
                <h3 class="panel-title">
                	Register Addr: 9600,904F - Clear Values
                </h3>
              </div>
              <div class="panel-body">
                <table class="table table-condensed">
                    <tr>
                      <td>
                        <button class="btn btn-primary" id="btn_set_9600_0">
                        Clear Test Pattern Register Value
                        </button>
                        &nbsp;&nbsp;&nbsp;&nbsp;
                        <button class="btn btn-primary" id="btn_set_904f_0">
                        Clear All Accumulated Counts
                        </button>
                        </td>
                    </tr>
                </table>
           	</div>
            </div>


            <div class="panel panel-default">
              <div class="panel-heading">
                <h3 class="panel-title">
                	Register Addr: 9601 - PRBS Test Pattern
                </h3>
              </div>
              <div class="panel-body">
                <table class="table table-condensed">
                    <tr>
                        <td>Enable</td>
                        <td>
                            <select style="width:120px"  id="reg_9601_14_val">
                            	<option value="0">DISABLE</option>
                            	<option value="1">ENABLE</option>
                            </select>
                        </td>
       <!--                <td>
                            <span class="pull-left">
                                <button class="btn btn-primary" id="btn_set_9601_14">
                                Set
                                </button>
                            	<button class="btn btn-success" id="btn_get_9601_14">
                            	Get
                            	</button>
                            </span>
                        </td> -->
                    </tr>
                    <tr>
                        <td>Keep_incoming_fs</td>
                        <td>
                            <select style="width:120px"  id="reg_9601_13_val">
                            	<option value="0">DISABLE</option>
                            	<option value="1">ENABLE</option>
                            </select>
                        </td>
      <!--                 <td>
                            <span class="pull-left">
                                <button class="btn btn-primary" id="btn_set_9601_13">
                                Set
                                </button>
                            	<button class="btn btn-success" id="btn_get_9601_13">
                            	Get
                            	</button>
                            </span>
                        </td> -->
                    </tr>

                    <tr>
                        <td>Channel select</td>
                        <td>
							<!-- [11]:1:FramerD, 0:NotSelected
							[10]:1:FramerC, 0:NotSelected
							[9]:1:FramerB, 0:NotSelected
							[8]:1:FramerA, 0:NotSelected -->
							<input class="my_checkbox" type="checkbox" id="FramerD">
							FramerD
							<input class="my_checkbox" type="checkbox" id="FramerC">
							FramerC
							<input class="my_checkbox" type="checkbox" id="FramerB">
							FramerB
							<input class="my_checkbox" type="checkbox" id="FramerA">
							FramerA
                        </td>
<!--                       <td>
                            <span class="pull-left">
                                <button class="btn btn-primary" id="btn_set_9601_12_to_8">
                                Set
                                </button>
                            	<button class="btn btn-success" id="btn_get_9601_12_to_8">
                            	Get
                            	</button>
                            </span>
                        </td> -->
                    </tr>

                    <tr>
                        <td>Direction (Checker)</td>
                        <td>
							<!-- "Direction (Checker)
							[7]: 1:Egress, 0:None
							[6]: 1:Ingress, 0:None" -->
							<input class="my_checkbox" type="checkbox" id="reg_9601_7_to_6_Egress">
							Egress
							<input class="my_checkbox" type="checkbox" id="reg_9601_7_to_6_Ingress">
							Ingress
                        </td>
<!--                       <td>
                            <span class="pull-left">
                                <button class="btn btn-primary" id="btn_set_9601_7_to_6">
                                Set
                                </button>
                            	<button class="btn btn-success" id="btn_get_9601_7_to_6">
                            	Get
                            	</button>
                            </span>
                        </td> -->
                    </tr>


                    <tr>
                        <td>Direction (Generator)</td>
                        <td>
							<!-- "Direction (Checker)
							[7]: 1:Egress, 0:None
							[6]: 1:Ingress, 0:None" -->
							<input class="my_checkbox" type="checkbox" id="reg_9601_5_to_4_Egress">
							Egress
							<input class="my_checkbox" type="checkbox" id="reg_9601_5_to_4_Ingress">
							Ingress
                        </td>
 <!--                      <td>
                            <span class="pull-left">
                                <button class="btn btn-primary" id="btn_set_9601_5_to_4">
                                Set
                                </button>
                            	<button class="btn btn-success" id="btn_get_9601_5_to_4">
                            	Get
                            	</button>
                            </span>
                        </td> -->
                    </tr>

          			<tr>
                        <td>Signal Type</td>
                        <td>
                        	<select style="width:120px"  id="reg_9601_3_to_0_val">
								<option value="0"> PRBS_7</option>
								<option value="1"> PRBS_9</option>
								<option value="2"> PRBS_11</option>
								<option value="3"> PRBS_15</option>
								<option value="4"> PRBS_20</option>
								<option value="5"> PRBS_23</option>
								<option value="6"> PRBS_29</option>
								<option value="7"> PRBS_31</option>
								<option value="8"> NULL</option>
								<option value="9"> AIS</option>
								<option value="10"> LCK</option>
								<option value="11"> OCI</option>
							</select>
                        </td>
      <!--                 <td>
                            <span class="pull-left">
                                <button class="btn btn-primary" id="btn_set_9601_3_to_0">
                                Set
                                </button>
                            	<button class="btn btn-success" id="btn_get_9601_3_to_0">
                            	Get
                            	</button>
                            </span>
                        </td> -->
                    </tr>

          			<tr>
                      <td colspan="3">
                            <span class="pull-left">
                                <button class="btn btn-primary" id="btn_set_9601_all">
                                Set
                                </button>
                                &nbsp;&nbsp;&nbsp;&nbsp;
                            	<button class="btn btn-success" id="btn_get_9601_all">
                            	Get
                            	</button>
                            </span>
                        </td>
                    </tr>

                </table>                

              </div>
            </div>
	</div>


	<div class="col-md-6">

        <div class="panel panel-default">
          <div class="panel-heading">
            <h3 class="panel-title">
            	Register Addr: 9602 - Pcs Test Pattern
            </h3>
          </div>
          <div class="panel-body">
            <table class="table table-condensed">
                <tr>
                    <td>Enable</td>
                    <td>
                        <select style="width:120px"  id="reg_9602_14_val">
                        	<option value="0">DISABLE</option>
                        	<option value="1">ENABLE</option>
                        </select>
                    </td>
<!--                   <td>
                        <span class="pull-left">
                            <button class="btn btn-primary" id="btn_set_9602_14">
                            Set
                            </button>
						<button class="btn btn-success" id="btn_get_9602_14">
							Get
							</button>
                        </span>
                    </td> -->
                </tr>

                <tr>
                    <td>Channel select</td>
                    <td>
						<!-- "Channel select, 1 means select
						[12]:1:FramerX00GE, 0:NotSelected
						[11]:1:FramerD, 0:NotSelected
						[10]:1:FramerC, 0:NotSelected
						[9]:1:FramerB, 0:NotSelected
						[8]:1:FramerA, 0:NotSelected"
 -->
						<input class="my_checkbox" type="checkbox" id="reg_9602_12_to_8_FramerX00GE">
						FramerX00GE
						<input class="my_checkbox" type="checkbox" id="reg_9602_12_to_8_FramerD">
						FramerD
						<input class="my_checkbox" type="checkbox" id="reg_9602_12_to_8_FramerC">
						FramerC
						<input class="my_checkbox" type="checkbox" id="reg_9602_12_to_8_FramerB">
						FramerB
						<input class="my_checkbox" type="checkbox" id="reg_9602_12_to_8_FramerA">
						FramerA
                    </td>
    <!--               <td>
                        <span class="pull-left">
                            <button class="btn btn-primary" id="btn_set_9602_12_to_8">
                            Set
                            </button>
                        	<button class="btn btn-success" id="btn_get_9602_12_to_8">
                        	Get
                        	</button>
                        </span>
                    </td> -->
                </tr>

                <tr>
                    <td>Direction (Checker)</td>
                    <td>
						<!-- "Direction (Checker)
						[7]: 1:Egress, 0:None
						[6]: 1:Ingress, 0:None" -->
						<input class="my_checkbox" type="checkbox" id="reg_9602_7_to_6_Egress">
						Egress
						<input class="my_checkbox" type="checkbox" id="reg_9602_7_to_6_Ingress">
						Ingress
                    </td>
 <!--                  <td>
                        <span class="pull-left">
                            <button class="btn btn-primary" id="btn_set_9602_7_to_6">
                            Set
                            </button>
                        	<button class="btn btn-success" id="btn_get_9602_7_to_6">
                        	Get
                        	</button>
                        </span>
                    </td> -->
                </tr>

                <tr>
                    <td>Direction (Generator)</td>
                    <td>
						<!-- "Direction (Checker)
						[7]: 1:Egress, 0:None
						[6]: 1:Ingress, 0:None" -->
						<input class="my_checkbox" type="checkbox" id="reg_9602_5_to_4_Egress">
						Egress
						<input class="my_checkbox" type="checkbox" id="reg_9602_5_to_4_Ingress">
						Ingress
                    </td>
   <!--                <td>
                        <span class="pull-left">
                            <button class="btn btn-primary" id="btn_set_9602_5_to_4">
                            Set
                            </button>
                        	<button class="btn btn-success" id="btn_get_9602_5_to_4">
                        	Get
                        	</button>
                        </span>
                    </td> -->
                </tr>

      			<tr>
                    <td>Signal Type</td>
                    <td>
                    	<select style="width:120px"  id="reg_9602_3_to_0_val">
							<option value="0"> IDLE</option>
							<option value="1"> LOCAL_FAULT</option>
							<option value="2"> REMOTE_FAULT</option>
						</select>
                    </td>
 <!--                  <td>
                        <span class="pull-left">
                            <button class="btn btn-primary" id="btn_set_9602_3_to_0">
                            Set
                            </button>
                        	<button class="btn btn-success" id="btn_get_9602_3_to_0">
                        	Get
                        	</button>
                        </span>
                    </td> -->
                </tr>
      			<tr>
                  <td colspan="3">
                        <span class="pull-left">
                            <button class="btn btn-primary" id="btn_set_9602_all">
                            Set
                            </button>
                            &nbsp;&nbsp;&nbsp;&nbsp;
                        	<button class="btn btn-success" id="btn_get_9602_all">
                        	Get
                        	</button>
                        </span>
                    </td>
                </tr>

            </table>                

          </div>
        </div>

        <div class="panel panel-default hide">
          <div class="panel-heading">
            <h3 class="panel-title">
            	Register Addr: 9603 - CoreCfec Test Pattern
            </h3>
          </div>
          <div class="panel-body">
            <table class="table table-condensed">

                <tr>
                    <td>Enable (Checker)</td>
                    <td>
                        <select style="width:120px"  id="reg_9603_5_val">
                        	<option value="0">DISABLE</option>
                        	<option value="1">ENABLE</option>
                        </select>
                    </td>
<!--                   <td>
                        <span class="pull-left">
                            <button class="btn btn-primary" id="btn_set_9603_5">
                            Set
                            </button>
                        	<button class="btn btn-success" id="btn_get_9603_5">
                        	Get
                        	</button>
                        </span>
                    </td> -->
                </tr>

                <tr>
                    <td>Enable (Generator)</td>
                    <td>
                        <select style="width:120px"  id="reg_9603_4_val">
                        	<option value="0">DISABLE</option>
                        	<option value="1">ENABLE</option>
                        </select>
                    </td>
<!--                   <td>
                        <span class="pull-left">
                            <button class="btn btn-primary" id="btn_set_9603_4">
                            Set
                            </button>
                        	<button class="btn btn-success" id="btn_get_9603_4">
                        	Get
                        	</button>
                        </span>
                    </td> -->
                </tr>

      			<tr>
                    <td>Signal Type</td>
                    <td>
						<!-- "Signal Type, (max: 6, invalid value: keep old setting)
						0: PRBS_7(default)
						1: PRBS_9
						2: PRBS_11
						3: PRBS_13
						4: PRBS_15
						5: PRBS_23
						6: PRBS_31" -->
                    	<select style="width:120px"  id="reg_9603_3_to_0_val">
							<option value="0"> PRBS_7</option>
							<option value="1"> PRBS_9</option>
							<option value="2"> PRBS_11</option>
							<option value="3"> PRBS_13</option>
							<option value="4"> PRBS_15</option>
							<option value="5"> PRBS_23</option>
							<option value="6"> PRBS_31</option>
						</select>
                    </td>
   <!--                <td>
                        <span class="pull-left">
                            <button class="btn btn-primary" id="btn_set_9603_3_to_0">
                            Set
                            </button>
                        	<button class="btn btn-success" id="btn_get_9603_3_to_0">
                        	Get
                        	</button>
                        </span>
                    </td> -->
                </tr>

      			<tr>
                  <td colspan="3">
                        <span class="pull-left">
                            <button class="btn btn-primary" id="btn_set_9603_all">
                            Set
                            </button>
                            &nbsp;&nbsp;&nbsp;&nbsp;
                        	<button class="btn btn-success" id="btn_get_9603_all">
                        	Get
                        	</button>
                        </span>
                    </td>
                </tr>
            </table>                

          </div>
        </div>


        <div class="panel panel-default">
          <div class="panel-heading">
            <h3 class="panel-title">
                Statistics
            </h3>
          </div>
          <div class="panel-body">

            <table class="table table-condensed">
                <tr>
                    <td width="42%">Uncorrected Count Accumulated</td>
                    <td>                        
                        <span id="uca" style="color:blue;font-size: 12px">
                        ---
                        </span>
                    </td>
                </tr>
            </table>

            <table class="table table-condensed">
                <tr>
                    <td width="42%">Register Name</td>
                    <td>Bit_Count</td>
                    <td>Bit_Error_Count</td>
                    <!-- <td>Opt.</td> -->
                </tr>
                <tr>
                    <td>PRBS/PCS Statistics Ingress</td>
                    <td>
                        <span id="ppsi_bit_count" style="color:blue;font-size: 12px">
                        ---
                        </span>
                    </td>
                    <td>
                        <span id="ppsi_bit_error_count" style="color:blue;font-size: 12px">
                        ---
                        </span>
                    </td>

<!--                     <td>
                        <span class="pull-left">
                            <button class="btn btn-success" id="btn_get_statistics1">
                            Get
                            </button>
                        </span>
                    </td> -->
                </tr>
                <tr>
                    <td>PRBS/PCS Statistics Egress</td>
                    <td>
                        <span id="ppse_bit_count" style="color:blue;font-size: 12px">
                        ---
                        </span>
                    </td>
                    <td>
                        <span id="ppse_bit_error_count" style="color:blue;font-size: 12px">
                        ---
                        </span>
                    </td>
  <!--                   <td>
                        <span class="pull-left">
                            <button class="btn btn-success" id="btn_get_statistics2">
                            Get
                            </button>
                        </span>
                    </td> -->
                </tr>

                <tr>
                  <td colspan="3">
                        <span class="pull-left">
                            <button class="btn btn-success" id="btn_get_statistics_all">
                            Get
                            </button>
                        </span>
                    </td>
                </tr>
            </table>                

          </div>
        </div>


	</div>


	<br>
	<br>

	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script type="text/javascript">
		function check_connect_status()
		{
			$("#info_bar").hide();
			url = "cgi/cgi_host.php?opt=check_connect_status";
			$.get(url, function(data, status){
				//console.log(data);
				if(data == 'connect_error')
				{
					$("#info_bar_text").html("Please check COM port connectivity ...");
					$("#info_bar").show();
				}

			});
		}

		//9601
		function btn_get_9601_14()
		{
			console.log("btn_get_9601_14...");
			url = "cgi/cgi_prbs1.php?opt=btn_get_9601_14";
			$.get(url, function(data, status){
				console.log(data);
				$('#reg_9601_14_val').val( data ).prop('selected',true);

			});
		}

		function btn_get_9601_13()
		{
			console.log("btn_get_9601_13...");
			url = "cgi/cgi_prbs1.php?opt=btn_get_9601_13";
			$.get(url, function(data, status){
				console.log(data);
				$('#reg_9601_13_val').val( data ).prop('selected',true);

			});
		}

		function btn_get_9601_12_to_8()
		{
			console.log("btn_get_9601_12_to_8...");
			url = "cgi/cgi_prbs1.php?opt=btn_get_9601_12_to_8";
			$.get(url, function(data, status){
				console.log(data);
				d=data.split('_');
				if(d[0] == 1)
					$("#FramerD").attr("checked", true);
				else
					$("#FramerD").attr("checked", false);
		
				if(d[1] == 1)
					$("#FramerC").attr("checked", true);
				else
					$("#FramerC").attr("checked", false);

				if(d[2] == 1)
					$("#FramerB").attr("checked", true);
				else
					$("#FramerB").attr("checked", false);

				if(d[3] == 1)
					$("#FramerA").attr("checked", true);
				else
					$("#FramerA").attr("checked", false);
			});
		}

		function btn_get_9601_7_to_6()
		{
			console.log("btn_get_9601_7_to_6...");
			url = "cgi/cgi_prbs1.php?opt=btn_get_9601_7_to_6";
			$.get(url, function(data, status){
				console.log(data);
				d=data.split('_');
				if(d[0] == 1)
					$("#reg_9601_7_to_6_Egress").attr("checked", true);
				else
					$("#reg_9601_7_to_6_Egress").attr("checked", false);
		
				if(d[1] == 1)
					$("#reg_9601_7_to_6_Ingress").attr("checked", true);
				else
					$("#reg_9601_7_to_6_Ingress").attr("checked", false);

			});
		}

		function btn_get_9601_5_to_4()
		{
			console.log("btn_get_9601_5_to_4...");
			url = "cgi/cgi_prbs1.php?opt=btn_get_9601_5_to_4";
			$.get(url, function(data, status){
				console.log(data);
				d=data.split('_');
				if(d[0] == 1)
					$("#reg_9601_5_to_4_Egress").attr("checked", true);
				else
					$("#reg_9601_5_to_4_Egress").attr("checked", false);
		
				if(d[1] == 1)
					$("#reg_9601_5_to_4_Ingress").attr("checked", true);
				else
					$("#reg_9601_5_to_4_Ingress").attr("checked", false);

			});
		}

		function btn_get_9601_3_to_0()
		{
			console.log("btn_get_9601_3_to_0...");
			url = "cgi/cgi_prbs1.php?opt=btn_get_9601_3_to_0";
			$.get(url, function(data, status){
				console.log(data);
				$('#reg_9601_3_to_0_val').val( data ).prop('selected',true);

			});
		}

	//9602
	function btn_get_9602_14(){
		console.log("btn_get_9602_14...");
		url = "cgi/cgi_prbs1.php?opt=btn_get_9602_14";
		$.get(url, function(data, status){
			console.log(data);
			$('#reg_9602_14_val').val( data ).prop('selected',true);

		});
	}

	function btn_get_9602_12_to_8(){
		console.log("btn_get_9602_12_to_8...");
		url = "cgi/cgi_prbs1.php?opt=btn_get_9602_12_to_8";
		$.get(url, function(data, status){
			console.log(data);
			d=data.split('_');

			if(d[0] == 1)
				$("#reg_9602_12_to_8_FramerX00GE").attr("checked", true);
			else
				$("#reg_9602_12_to_8_FramerX00GE").attr("checked", false);

			if(d[1] == 1)
				$("#reg_9602_12_to_8_FramerD").attr("checked", true);
			else
				$("#reg_9602_12_to_8_FramerD").attr("checked", false);
	
			if(d[2] == 1)
				$("#reg_9602_12_to_8_FramerC").attr("checked", true);
			else
				$("#reg_9602_12_to_8_FramerC").attr("checked", false);

			if(d[3] == 1)
				$("#reg_9602_12_to_8_FramerB").attr("checked", true);
			else
				$("#reg_9602_12_to_8_FramerB").attr("checked", false);

			if(d[4] == 1)
				$("#reg_9602_12_to_8_FramerA").attr("checked", true);
			else
				$("#reg_9602_12_to_8_FramerA").attr("checked", false);
		});
	}

	function btn_get_9602_7_to_6(){
		console.log("btn_get_9602_7_to_6...");
		url = "cgi/cgi_prbs1.php?opt=btn_get_9602_7_to_6";
		$.get(url, function(data, status){
			console.log(data);
			d=data.split('_');
			if(d[0] == 1)
				$("#reg_9602_7_to_6_Egress").attr("checked", true);
			else
				$("#reg_9602_7_to_6_Egress").attr("checked", false);
	
			if(d[1] == 1)
				$("#reg_9602_7_to_6_Ingress").attr("checked", true);
			else
				$("#reg_9602_7_to_6_Ingress").attr("checked", false);

		});
	}

	function btn_get_9602_5_to_4(){
		console.log("btn_get_9602_5_to_4...");
		url = "cgi/cgi_prbs1.php?opt=btn_get_9602_5_to_4";
		$.get(url, function(data, status){
			console.log(data);
			d=data.split('_');
			if(d[0] == 1)
				$("#reg_9602_5_to_4_Egress").attr("checked", true);
			else
				$("#reg_9602_5_to_4_Egress").attr("checked", false);
	
			if(d[1] == 1)
				$("#reg_9602_5_to_4_Ingress").attr("checked", true);
			else
				$("#reg_9602_5_to_4_Ingress").attr("checked", false);

		});
	}

	function btn_get_9602_3_to_0(){
		console.log("btn_get_9602_3_to_0...");
		url = "cgi/cgi_prbs1.php?opt=btn_get_9602_3_to_0";
		$.get(url, function(data, status){
			console.log(data);
			$('#reg_9602_3_to_0_val').val( data ).prop('selected',true);

		});
	}



    //Statistics
    function btn_get_statistics1(){
        console.log("btn_get_statistics1...");
        url = "cgi/cgi_prbs1.php?opt=btn_get_statistics1";
        $.get(url, function(data, status){
            console.log(data);
            d=data.split('_');
            $('#ppsi_bit_count').html( d[0] );
            $('#ppsi_bit_error_count').html( d[1] );
        });
    }

    function btn_get_statistics2(){
        console.log("btn_get_statistics2...");
        url = "cgi/cgi_prbs1.php?opt=btn_get_statistics2";
        $.get(url, function(data, status){
            console.log(data);
            d=data.split('_');
            $('#ppse_bit_count').html( d[0] );
            $('#ppse_bit_error_count').html( d[1] );
        });
    }

    function btn_get_uca(){
        console.log("btn_get_uca...");
        url = "cgi/cgi_prbs1.php?opt=btn_get_uca";
        $.get(url, function(data, status){
            console.log(data);
            // d=data.split('_');
            $('#uca').html( data );
        });
    }



		$(document).ready(function(){
			check_connect_status();
			$("#info_bar").hide();

			//9600-------------------------------------------------------------------------------
			$("#btn_set_9600_0").click(function(){
				console.log("btn_set_9600_0...");
				url = "cgi/cgi_prbs1.php?opt=btn_set_9600_0";
				$.get(url, function(data, status){
					console.log(data);
				});
			});

            $("#btn_set_904f_0").click(function(){
                console.log("btn_set_904f_0...");
                url = "cgi/cgi_prbs1.php?opt=btn_set_904f_0";
                $.get(url, function(data, status){
                    console.log(data);
                });
            });



			//9601--------------------------------------------------------------------------------
			$("#btn_get_9601_14").click(function(){
					btn_get_9601_14();
			});
			$("#btn_set_9601_14").click(function(){
				var reg_9601_14_val =  $("#reg_9601_14_val").val();
				console.log("btn_set_9601_14...");
				url = "cgi/cgi_prbs1.php?opt=btn_set_9601_14" + "&reg_9601_14_val=" + reg_9601_14_val;
				$.get(url, function(data, status){
					console.log(data);
				});
			});


			$("#btn_get_9601_13").click(function(){
				btn_get_9601_13();
			});
			$("#btn_set_9601_13").click(function(){
				var reg_9601_13_val =  $("#reg_9601_13_val").val();
				console.log("btn_set_9601_13...");
				url = "cgi/cgi_prbs1.php?opt=btn_set_9601_13" + "&reg_9601_13_val=" + reg_9601_13_val;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_get_9601_12_to_8").click(function(){
				btn_get_9601_12_to_8();
			});
			$("#btn_set_9601_12_to_8").click(function(){
				if($("#FramerD").prop("checked") == true) FramerD = '1'; else FramerD = '0';
				if($("#FramerC").prop("checked") == true) FramerC = '1'; else FramerC = '0';
				if($("#FramerB").prop("checked") == true) FramerB = '1'; else FramerB = '0';
				if($("#FramerA").prop("checked") == true) FramerA = '1'; else FramerA = '0';

				reg_9601_12_to_8_val = FramerD+'_'+FramerC+'_'+FramerB+'_'+FramerA;
				console.log(reg_9601_12_to_8_val);

				console.log("btn_set_9601_12_to_8...");
				url = "cgi/cgi_prbs1.php?opt=btn_set_9601_12_to_8" + "&reg_9601_12_to_8_val=" + reg_9601_12_to_8_val;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_get_9601_7_to_6").click(function(){
				btn_get_9601_7_to_6();
			});
			$("#btn_set_9601_7_to_6").click(function(){
				if($("#reg_9601_7_to_6_Egress").prop("checked") == true) reg_9601_7_to_6_Egress = '1'; else reg_9601_7_to_6_Egress = '0';

				if($("#reg_9601_7_to_6_Ingress").prop("checked") == true) reg_9601_7_to_6_Ingress = '1'; else reg_9601_7_to_6_Ingress = '0';

				reg_9601_7_to_6_val = reg_9601_7_to_6_Egress+'_'+reg_9601_7_to_6_Ingress;
				console.log(reg_9601_7_to_6_val);

				console.log("btn_set_9601_7_to_6...");
				url = "cgi/cgi_prbs1.php?opt=btn_set_9601_7_to_6" + "&reg_9601_7_to_6_val=" + reg_9601_7_to_6_val;
				$.get(url, function(data, status){
					console.log(data);
				});
			});


			$("#btn_get_9601_5_to_4").click(function(){
				btn_get_9601_5_to_4();
			});
			$("#btn_set_9601_5_to_4").click(function(){
				if($("#reg_9601_5_to_4_Egress").prop("checked") == true) reg_9601_5_to_4_Egress = '1'; else reg_9601_5_to_4_Egress = '0';

				if($("#reg_9601_5_to_4_Ingress").prop("checked") == true) reg_9601_5_to_4_Ingress = '1'; else reg_9601_5_to_4_Ingress = '0';

				reg_9601_5_to_4_val = reg_9601_5_to_4_Egress+'_'+reg_9601_5_to_4_Ingress;
				console.log(reg_9601_5_to_4_val);

				console.log("btn_set_9601_5_to_4...");
				url = "cgi/cgi_prbs1.php?opt=btn_set_9601_5_to_4" + "&reg_9601_5_to_4_val=" + reg_9601_5_to_4_val;
				$.get(url, function(data, status){
					console.log(data);
				});
			});


			$("#btn_get_9601_3_to_0").click(function(){
				btn_get_9601_3_to_0();
			});
			$("#btn_set_9601_3_to_0").click(function(){
				var reg_9601_3_to_0_val =  $("#reg_9601_3_to_0_val").val();
				console.log("btn_set_9601_3_to_0...");
				console.log(reg_9601_3_to_0_val);
				url = "cgi/cgi_prbs1.php?opt=btn_set_9601_3_to_0" + "&reg_9601_3_to_0_val=" + reg_9601_3_to_0_val;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			//9602--------------------------------------------------------------------------------
			$("#btn_get_9602_14").click(function(){
				btn_get_9602_14();
			});
			$("#btn_set_9602_14").click(function(){
				var reg_9602_14_val =  $("#reg_9602_14_val").val();
				console.log("btn_set_9602_14...");
				url = "cgi/cgi_prbs1.php?opt=btn_set_9602_14" + "&reg_9602_14_val=" + reg_9602_14_val;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_get_9602_12_to_8").click(function(){
				btn_get_9602_12_to_8();
			});
			$("#btn_set_9602_12_to_8").click(function(){
				if($("#reg_9602_12_to_8_FramerX00GE").prop("checked") == true) FramerX00GE = '1'; else FramerX00GE = '0';
				if($("#reg_9602_12_to_8_FramerD").prop("checked") == true) FramerD = '1'; else FramerD = '0';
				if($("#reg_9602_12_to_8_FramerC").prop("checked") == true) FramerC = '1'; else FramerC = '0';
				if($("#reg_9602_12_to_8_FramerB").prop("checked") == true) FramerB = '1'; else FramerB = '0';
				if($("#reg_9602_12_to_8_FramerA").prop("checked") == true) FramerA = '1'; else FramerA = '0';

				reg_9602_12_to_8_val = FramerX00GE +'_'+ FramerD+'_'+FramerC+'_'+FramerB+'_'+FramerA;
				console.log(reg_9602_12_to_8_val);

				console.log("btn_set_9602_12_to_8...");
				url = "cgi/cgi_prbs1.php?opt=btn_set_9602_12_to_8" + "&reg_9602_12_to_8_val=" + reg_9602_12_to_8_val;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_get_9602_7_to_6").click(function(){
				btn_get_9602_7_to_6();
			});
			$("#btn_set_9602_7_to_6").click(function(){
				if($("#reg_9602_7_to_6_Egress").prop("checked") == true) reg_9602_7_to_6_Egress = '1'; else reg_9602_7_to_6_Egress = '0';

				if($("#reg_9602_7_to_6_Ingress").prop("checked") == true) reg_9602_7_to_6_Ingress = '1'; else reg_9602_7_to_6_Ingress = '0';

				reg_9602_7_to_6_val = reg_9602_7_to_6_Egress+'_'+reg_9602_7_to_6_Ingress;
				console.log(reg_9602_7_to_6_val);

				console.log("btn_set_9602_7_to_6...");
				url = "cgi/cgi_prbs1.php?opt=btn_set_9602_7_to_6" + "&reg_9602_7_to_6_val=" + reg_9602_7_to_6_val;
				$.get(url, function(data, status){
					console.log(data);
				});
			});


			$("#btn_get_9602_5_to_4").click(function(){
				btn_get_9602_5_to_4();
			});
			$("#btn_set_9602_5_to_4").click(function(){
				if($("#reg_9602_5_to_4_Egress").prop("checked") == true) reg_9602_5_to_4_Egress = '1'; else reg_9602_5_to_4_Egress = '0';

				if($("#reg_9602_5_to_4_Ingress").prop("checked") == true) reg_9602_5_to_4_Ingress = '1'; else reg_9602_5_to_4_Ingress = '0';


				reg_9602_5_to_4_val = reg_9602_5_to_4_Egress+'_'+reg_9602_5_to_4_Ingress;
				console.log(reg_9602_5_to_4_val);

				console.log("btn_set_9602_5_to_4...");
				url = "cgi/cgi_prbs1.php?opt=btn_set_9602_5_to_4" + "&reg_9602_5_to_4_val=" + reg_9602_5_to_4_val;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_get_9602_3_to_0").click(function(){
				btn_get_9602_3_to_0();
			});
			$("#btn_set_9602_3_to_0").click(function(){
				var reg_9602_3_to_0_val =  $("#reg_9602_3_to_0_val").val();
				console.log("btn_set_9602_3_to_0...");
				console.log(reg_9602_3_to_0_val);
				url = "cgi/cgi_prbs1.php?opt=btn_set_9602_3_to_0" + "&reg_9602_3_to_0_val=" + reg_9602_3_to_0_val;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			//9603
			$("#btn_get_9603_5").click(function(){
					console.log("btn_get_9603_5...");
					url = "cgi/cgi_prbs1.php?opt=btn_get_9603_5";
					$.get(url, function(data, status){
						console.log(data);
						$('#reg_9603_5_val').val( data ).prop('selected',true);

					});
				});

			$("#btn_set_9603_5").click(function(){
				var reg_9603_5_val =  $("#reg_9603_5_val").val();
				console.log("btn_set_9603_5...");
				url = "cgi/cgi_prbs1.php?opt=btn_set_9603_5" + "&reg_9603_5_val=" + reg_9603_5_val;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_get_9603_4").click(function(){
					console.log("btn_get_9603_4...");
					url = "cgi/cgi_prbs1.php?opt=btn_get_9603_4";
					$.get(url, function(data, status){
						console.log(data);
						$('#reg_9603_4_val').val( data ).prop('selected',true);

					});
				});

			$("#btn_set_9603_4").click(function(){
				var reg_9603_4_val =  $("#reg_9603_4_val").val();
				console.log("btn_set_9603_4...");
				url = "cgi/cgi_prbs1.php?opt=btn_set_9603_4" + "&reg_9603_4_val=" + reg_9603_4_val;
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_get_9603_3_to_0").click(function(){
					console.log("btn_get_9603_3_to_0...");
					url = "cgi/cgi_prbs1.php?opt=btn_get_9603_3_to_0";
					$.get(url, function(data, status){
						console.log(data);
						$('#reg_9603_3_to_0_val').val( data ).prop('selected',true);

					});
				});

			$("#btn_set_9603_3_to_0").click(function(){
				var reg_9603_3_to_0_val =  $("#reg_9603_3_to_0_val").val();
				console.log("btn_set_9603_3_to_0...");
				console.log(reg_9603_3_to_0_val);
				url = "cgi/cgi_prbs1.php?opt=btn_set_9603_3_to_0" + "&reg_9603_3_to_0_val=" + reg_9603_3_to_0_val;
				$.get(url, function(data, status){
					console.log(data);
				});
			});


			//-----------------------------------------------------------------------------
			//9601
			$("#btn_set_9601_all").click(function(){
				//prepare params ...
				var reg_9601_14_val =  $("#reg_9601_14_val").val();
				var reg_9601_13_val =  $("#reg_9601_13_val").val();

				if($("#FramerD").prop("checked") == true) FramerD = '1'; else FramerD = '0';
				if($("#FramerC").prop("checked") == true) FramerC = '1'; else FramerC = '0';
				if($("#FramerB").prop("checked") == true) FramerB = '1'; else FramerB = '0';
				if($("#FramerA").prop("checked") == true) FramerA = '1'; else FramerA = '0';
				var reg_9601_12_to_8_val = '0'+ FramerD + FramerC + FramerB + FramerA

				if($("#reg_9601_7_to_6_Egress").prop("checked") == true) reg_9601_7_to_6_Egress = '1'; else reg_9601_7_to_6_Egress = '0';
				if($("#reg_9601_7_to_6_Ingress").prop("checked") == true) reg_9601_7_to_6_Ingress = '1'; else reg_9601_7_to_6_Ingress = '0';
				var reg_9601_7_to_6_val = reg_9601_7_to_6_Egress + reg_9601_7_to_6_Ingress

				if($("#reg_9601_5_to_4_Egress").prop("checked") == true) reg_9601_5_to_4_Egress = '1'; else reg_9601_5_to_4_Egress = '0';
				if($("#reg_9601_5_to_4_Ingress").prop("checked") == true) reg_9601_5_to_4_Ingress = '1'; else reg_9601_5_to_4_Ingress = '0';
				var reg_9601_5_to_4_val = reg_9601_5_to_4_Egress + reg_9601_5_to_4_Ingress

				var reg_9601_3_to_0_val = (parseInt($("#reg_9601_3_to_0_val").val())).toString(2).padStart(4 , '0')
		
				reg_9601_val = '0'+reg_9601_14_val+reg_9601_13_val+reg_9601_12_to_8_val+reg_9601_7_to_6_val+reg_9601_5_to_4_val+reg_9601_3_to_0_val

				//reg_9601_val
				console.log("btn_set_9601_all...");
				console.log(reg_9601_val);

				url = "cgi/cgi_prbs1.php?opt=btn_set_9601_all" + "&reg_9601_val=" + parseInt(reg_9601_val,2);
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_get_9601_all").click(function(){
				btn_get_9601_14();
				btn_get_9601_13();
				btn_get_9601_12_to_8();
				btn_get_9601_7_to_6();
				btn_get_9601_5_to_4();
				btn_get_9601_3_to_0();
			});

			//9602---------------------------------------------------------------------------
			$("#btn_set_9602_all").click(function(){
				//prepare params ...
				var reg_9602_14_val =  $("#reg_9602_14_val").val();
				var reg_9602_13_val =  '0';

				if($("#reg_9602_12_to_8_FramerX00GE").prop("checked") == true) FramerX00GE = '1'; else FramerX00GE = '0';
				if($("#reg_9602_12_to_8_FramerD").prop("checked") == true) FramerD = '1'; else FramerD = '0';
				if($("#reg_9602_12_to_8_FramerC").prop("checked") == true) FramerC = '1'; else FramerC = '0';
				if($("#reg_9602_12_to_8_FramerB").prop("checked") == true) FramerB = '1'; else FramerB = '0';
				if($("#reg_9602_12_to_8_FramerA").prop("checked") == true) FramerA = '1'; else FramerA = '0';
				var reg_9602_12_to_8_val = FramerX00GE + FramerD + FramerC + FramerB + FramerA

				if($("#reg_9602_7_to_6_Egress").prop("checked") == true) reg_9602_7_to_6_Egress = '1'; else reg_9602_7_to_6_Egress = '0';
				if($("#reg_9602_7_to_6_Ingress").prop("checked") == true) reg_9602_7_to_6_Ingress = '1'; else reg_9602_7_to_6_Ingress = '0';
				var reg_9602_7_to_6_val = reg_9602_7_to_6_Egress + reg_9602_7_to_6_Ingress

				if($("#reg_9602_5_to_4_Egress").prop("checked") == true) reg_9602_5_to_4_Egress = '1'; else reg_9602_5_to_4_Egress = '0';
				if($("#reg_9602_5_to_4_Ingress").prop("checked") == true) reg_9602_5_to_4_Ingress = '1'; else reg_9602_5_to_4_Ingress = '0';
				var reg_9602_5_to_4_val = reg_9602_5_to_4_Egress + reg_9602_5_to_4_Ingress

				var reg_9602_3_to_0_val = (parseInt($("#reg_9602_3_to_0_val").val())).toString(2).padStart(4 , '0')
		
				reg_9602_val = '0'+reg_9602_14_val+reg_9602_13_val+reg_9602_12_to_8_val+reg_9602_7_to_6_val+reg_9602_5_to_4_val+reg_9602_3_to_0_val

				//reg_9602_val
				console.log("btn_set_9602_all...");
				console.log(reg_9602_val);

				url = "cgi/cgi_prbs1.php?opt=btn_set_9602_all" + "&reg_9602_val=" + parseInt(reg_9602_val,2);
				$.get(url, function(data, status){
					console.log(data);
				});
			});

			$("#btn_get_9602_all").click(function(){
				btn_get_9602_14();
				// btn_get_9602_13();
				btn_get_9602_12_to_8();
				btn_get_9602_7_to_6();
				btn_get_9602_5_to_4();
				btn_get_9602_3_to_0();
			});

		//9602---------------------------------------------------------------------------
		$("#btn_set_9603_all").click(function(){
			//prepare params ...
			var reg_9603_15_to_6_val = '0000000000'
			var reg_9603_5_val =  $("#reg_9603_5_val").val();
			var reg_9603_4_val =  $("#reg_9603_4_val").val();
			var reg_9603_3_to_0_val = (parseInt($("#reg_9603_3_to_0_val").val())).toString(2).padStart(4 , '0')

			reg_9603_val = reg_9603_15_to_6_val+reg_9603_5_val+reg_9603_4_val+reg_9603_3_to_0_val;

			//reg_9603_val
			console.log("btn_set_9603_all...");
			console.log(reg_9603_val);

			url = "cgi/cgi_prbs1.php?opt=btn_set_9603_all" + "&reg_9603_val=" + parseInt(reg_9603_val,2);
			$.get(url, function(data, status){
				console.log(data);
			});
		});

		$("#btn_get_9603_all").click(function(){
			btn_get_9603_5();
			btn_get_9603_4();
			btn_get_9603_3_to_0();
		});


        //Statistics
        $("#btn_get_statistics1").click(function(){
            btn_get_statistics1();
        });
        $("#btn_get_statistics2").click(function(){
            btn_get_statistics2();
        });

        $("#btn_get_statistics_all").click(function(){
            btn_get_statistics1();
            btn_get_statistics2();

            btn_get_uca();
        });
        

	});
	</script>

</body>
</html>
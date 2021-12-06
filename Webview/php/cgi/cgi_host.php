<?php
	require_once("../php_python.php"); 
	//$str = "Test, php invoke python ok!";
	// $arrayName = array('aaa' => 'vaaa', 'bbb' => 'vbbb', 'ccc' => 'vccc' );
	// echo json_encode($arrayName);
	$opt = $_GET['opt'];
	#$ret = ppython("hello::echo", $str);
	// $ret = ppython("gpio::get_gpio_main");
	// echo $ret;

	switch ($opt)
	{
		case "check_connect_status":
			$ret = ppython("host::check_connect_status");
			echo $ret;
		  	break;

		/*power*/
		case "btn_get_cfpv":
			$cfpv_get_p1 = $_GET['cfpv_get_p1'];
			$ret = ppython("host::btn_get_cfpv", $cfpv_get_p1);
			echo $ret;
		  	break;
		case "btn_set_cfpv":
			$cfpv_set_p1 	= $_GET['cfpv_set_p1'];
			$ret = ppython("host::btn_set_cfpv", $cfpv_set_p1);
			echo $ret;
		  	break;
		case "btn_get_cfpi":
			$cfpi_get_p1 = $_GET['cfpi_get_p1'];
			$ret = ppython("host::btn_get_cfpi", $cfpi_get_p1);
			echo $ret;
		  	break;
		case "btn_get_cfpwr":
			$cfpwr_get_p1 = $_GET['cfpwr_get_p1'];
			$ret = ppython("host::btn_get_cfpwr", $cfpwr_get_p1);
			echo $ret;
		  	break;
		case "btn_get_cfpip":
			$ret = ppython("host::btn_get_cfpip");
			echo $ret;
		  	break;
		case "btn_set_cfpip":
			$cfpip_set_p1 	= $_GET['cfpip_set_p1'];
			$ret = ppython("host::btn_set_cfpip", $cfpip_set_p1);
			echo $ret;
		  	break;

		case "btn_get_cfpwroff":
			$ret = ppython("host::btn_get_cfpwroff");
			echo $ret;
		  	break;
		case "btn_set_cfpwroff":
			$cfpwroff_set_p1 	= $_GET['cfpwroff_set_p1'];
			$ret = ppython("host::btn_set_cfpwroff", $cfpwroff_set_p1);
			echo $ret;
		  	break;

		 /*mdio*/
		case "btn_get_mdd":
			$ret = ppython("host::btn_get_mdd");
			echo $ret;
		  	break;
		case "btn_set_mdd":
			$mdd_p1 	= $_GET['mdd_p1'];
			$ret = ppython("host::btn_set_mdd", $mdd_p1);
			echo $ret;
		  	break;
		case "btn_get_mdda":
			$mdda_p1 	= $_GET['mdda_p1'];
			$ret = ppython("host::btn_get_mdda", $mdda_p1);
			echo $ret;
		  	break;
		case "btn_set_mdda":
			$mdda_p1 	= $_GET['mdda_p1'];
			$ret = ppython("host::btn_set_mdda", $mdda_p1);
			echo $ret;
		  	break;
		case "btn_get_mdio":
			$mdio_p1 	= $_GET['mdio_p1'];
			$ret = ppython("host::btn_get_mdio", $mdio_p1);
			echo $ret;
		  	break;
		case "btn_set_mdio":
			$mdio_p1 	= $_GET['mdio_p1'];
			$mdio_p2 	= $_GET['mdio_p2'];
			$ret = ppython("host::btn_set_mdio", $mdio_p1, $mdio_p2);
			echo $ret;
		  	break;
		case "btn_set_mda":
			$mda_p1 	= $_GET['mda_p1'];
			$ret = ppython("host::btn_set_mda", $mda_p1);
			echo $ret;
		  	break;
		case "btn_get_mds":
			$ret = ppython("host::btn_get_mds");
			echo $ret;
		  	break;
		case "btn_set_mds":
			$mds_p1 	= $_GET['mds_p1'];
			$ret = ppython("host::btn_set_mds", $mds_p1);
			echo $ret;
		  	break;



		 /*msa pin*/
		case "get_msapin":
			$ret = ppython("host::get_msapin");
			echo json_encode($ret);
		  	break;
		case "set_msapin":
			$idx 	= $_POST['idx'];
			$val 	= $_POST['val'];
			$ret = ppython("host::set_msapin", $idx, $val);
			echo $ret;
		  	break;
		 /*other*/
		 case "btn_get_pcbatemp":
			$pcbatemp_get_p1 = $_GET['pcbatemp_get_p1'];
			$ret = ppython("host::btn_get_pcbatemp", $pcbatemp_get_p1);
			echo $ret;
		  	break;

		case "btn_get_jlink":
			$ret = ppython("host::btn_get_jlink");
			echo $ret;
		  	break;
		case "btn_set_jlink":
			$jlink_set_p1 	= $_GET['jlink_set_p1'];
			$ret = ppython("host::btn_set_jlink", $jlink_set_p1);
			echo $ret;
		  	break;
		case "btn_get_bmset":
			$bmset_get_p1 	= $_GET['bmset_get_p1'];
			$ret = ppython("host::btn_get_bmset", $bmset_get_p1);
			echo $ret;
		  	break;
		case "btn_set_bmset":
			$bmset_set_p1 	= $_GET['bmset_set_p1'];
			$bmset_set_p2 	= $_GET['bmset_set_p2'];
			$ret = ppython("host::btn_set_bmset", $bmset_set_p1, $bmset_set_p2);
			echo $ret;
		  	break;

		case "curr_state_txt_get":
			$ret = ppython("host::curr_state_txt_get");
			echo $ret;
		  	break;


		case "btn_get_fan_rate":
			$ret = ppython("host::btn_get_fan_rate");
			echo $ret;
		  	break;
		case "btn_set_fan_rate":
			$fan_rate_p1 	= $_GET['fan_rate_p1'];
			$ret = ppython("host::btn_set_fan_rate", $fan_rate_p1);
			echo $ret;
		  	break;

		//------------------------------------------------------------------------
		case "get_gpio1":
			$ret = ppython("host::get_gpio1");
			echo json_encode($ret);
		  	break;
		case "set_gpio1":
			$idx 	= $_POST['idx'];
			$val 	= $_POST['val'];
			$ret = ppython("host::set_gpio1", $idx, $val);
			echo $ret;
		  	break;
		case "get_gpio2":
			$ret = ppython("host::get_gpio2");
			echo json_encode($ret);
			break;
		case "set_gpio2":
			$idx 	= $_POST['idx'];
			$val 	= $_POST['val'];
			$ret = ppython("host::set_gpio2", $idx, $val);
			echo $ret;
		  	break;
		case "get_gpio3":
			$ret = ppython("host::get_gpio3");
			echo json_encode($ret);
			  break;	  	
		case "set_gpio3":
			$idx 	= $_POST['idx'];
			$val 	= $_POST['val'];
			$ret = ppython("host::set_gpio3", $idx, $val);
			echo $ret;
		  	break;

		case "write_password":
			$ret = ppython("host::write_password");
			echo $ret;
		  	break;



		default:
			echo "null";
	}

	//echo "100110";
?>
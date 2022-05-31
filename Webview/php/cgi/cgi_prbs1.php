<?php
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		//network size----------------------------------------------------------------------
		//0.
		// case "btn_get_lpb":
		// 	$ret = ppython("prbs::btn_get_lpb");
		// 	echo $ret;
		//   	break;
		// case "btn_set_lpb":
		// 	$lpb_status 	= $_GET['lpb_status'];
		// 	$ret = ppython("prbs::btn_set_lpb", $lpb_status);
		// 	echo $ret;
		// 	  break;
		//1.
		
		case "btn_set_904f_0":
			$ret = ppython("prbs1::btn_set_904f_0");
			echo $ret;
			break;

		//9600
		case "btn_set_9600_0":
			$ret = ppython("prbs1::btn_set_9600_0");
			echo $ret;
			break;
		//9601
		case "btn_get_9601_14":
			$ret = ppython("prbs1::btn_get_9601_14");
			echo $ret;
		  	break;
		case "btn_set_9601_14":
			$reg_9601_14_val 	= $_GET['reg_9601_14_val'];
			$ret = ppython("prbs1::btn_set_9601_14", $reg_9601_14_val);
			echo $ret;
			 break;

		case "btn_get_9601_13":
			$ret = ppython("prbs1::btn_get_9601_13");
			echo $ret;
		  	break;
		case "btn_set_9601_13":
			$reg_9601_13_val 	= $_GET['reg_9601_13_val'];
			$ret = ppython("prbs1::btn_set_9601_13", $reg_9601_13_val);
			echo $ret;
			 break;

		case "btn_get_9601_12_to_8":
			$ret = ppython("prbs1::btn_get_9601_12_to_8");
			echo $ret;
		  	break;

		case "btn_set_9601_12_to_8":
			$reg_9601_12_to_8_val 	= $_GET['reg_9601_12_to_8_val'];
			$ret = ppython("prbs1::btn_set_9601_12_to_8", $reg_9601_12_to_8_val);
			echo $ret;
			 break;


		case "btn_get_9601_7_to_6":
			$ret = ppython("prbs1::btn_get_9601_7_to_6");
			echo $ret;
		  	break;
		  	
		case "btn_set_9601_7_to_6":
			$reg_9601_7_to_6_val 	= $_GET['reg_9601_7_to_6_val'];
			$ret = ppython("prbs1::btn_set_9601_7_to_6", $reg_9601_7_to_6_val);
			echo $ret;
			 break;


		case "btn_get_9601_5_to_4":
			$ret = ppython("prbs1::btn_get_9601_5_to_4");
			echo $ret;
		  	break;
		  	
		case "btn_set_9601_5_to_4":
			$reg_9601_5_to_4_val 	= $_GET['reg_9601_5_to_4_val'];
			$ret = ppython("prbs1::btn_set_9601_5_to_4", $reg_9601_5_to_4_val);
			echo $ret;
			 break;

		case "btn_get_9601_3_to_0":
			$ret = ppython("prbs1::btn_get_9601_3_to_0");
			echo $ret;
		  	break;

		case "btn_set_9601_3_to_0":
			$reg_9601_3_to_0_val 	= $_GET['reg_9601_3_to_0_val'];
			$ret = ppython("prbs1::btn_set_9601_3_to_0", $reg_9601_3_to_0_val);
			echo $ret;
			 break;


		case "btn_set_9601_all":
			$reg_9601_val 	= $_GET['reg_9601_val'];
			$ret = ppython("prbs1::btn_set_9601_all", $reg_9601_val);
			echo $ret;
			 break;



		//9602
		case "btn_get_9602_14":
			$ret = ppython("prbs1::btn_get_9602_14");
			echo $ret;
		  	break;
		case "btn_set_9602_14":
			$reg_9602_14_val 	= $_GET['reg_9602_14_val'];
			$ret = ppython("prbs1::btn_set_9602_14", $reg_9602_14_val);
			echo $ret;
			 break;

		case "btn_get_9602_12_to_8":
				$ret = ppython("prbs1::btn_get_9602_12_to_8");
				echo $ret;
			  	break;

		case "btn_set_9602_12_to_8":
			$reg_9602_12_to_8_val 	= $_GET['reg_9602_12_to_8_val'];
			$ret = ppython("prbs1::btn_set_9602_12_to_8", $reg_9602_12_to_8_val);
			echo $ret;
			 break;

		case "btn_get_9602_7_to_6":
			$ret = ppython("prbs1::btn_get_9602_7_to_6");
			echo $ret;
		  	break;
		  	
		case "btn_set_9602_7_to_6":
			$reg_9602_7_to_6_val 	= $_GET['reg_9602_7_to_6_val'];
			$ret = ppython("prbs1::btn_set_9602_7_to_6", $reg_9602_7_to_6_val);
			echo $ret;
			 break;


		case "btn_get_9602_5_to_4":
			$ret = ppython("prbs1::btn_get_9602_5_to_4");
			echo $ret;
		  	break;
		  	
		case "btn_set_9602_5_to_4":
			$reg_9602_5_to_4_val 	= $_GET['reg_9602_5_to_4_val'];
			$ret = ppython("prbs1::btn_set_9602_5_to_4", $reg_9602_5_to_4_val);
			echo $ret;
			 break;

		case "btn_get_9602_3_to_0":
			$ret = ppython("prbs1::btn_get_9602_3_to_0");
			echo $ret;
		  	break;

		case "btn_set_9602_3_to_0":
			$reg_9602_3_to_0_val 	= $_GET['reg_9602_3_to_0_val'];
			$ret = ppython("prbs1::btn_set_9602_3_to_0", $reg_9602_3_to_0_val);
			echo $ret;
			 break;

		case "btn_set_9602_all":
			$reg_9602_val 	= $_GET['reg_9602_val'];
			$ret = ppython("prbs1::btn_set_9602_all", $reg_9602_val);
			echo $ret;
			 break;


		//9603
		case "btn_get_9603_5":
			$ret = ppython("prbs1::btn_get_9603_5");
			echo $ret;
		  	break;
		case "btn_set_9603_5":
			$reg_9603_5_val 	= $_GET['reg_9603_5_val'];
			$ret = ppython("prbs1::btn_set_9603_5", $reg_9603_5_val);
			echo $ret;
			 break;

		case "btn_get_9603_4":
			$ret = ppython("prbs1::btn_get_9603_4");
			echo $ret;
		  	break;
		case "btn_set_9603_4":
			$reg_9603_4_val 	= $_GET['reg_9603_4_val'];
			$ret = ppython("prbs1::btn_set_9603_4", $reg_9603_4_val);
			echo $ret;
			 break;

		case "btn_get_9603_3_to_0":
			$ret = ppython("prbs1::btn_get_9603_3_to_0");
			echo $ret;
		  	break;

		case "btn_set_9603_3_to_0":
			$reg_9603_3_to_0_val 	= $_GET['reg_9603_3_to_0_val'];
			$ret = ppython("prbs1::btn_set_9603_3_to_0", $reg_9603_3_to_0_val);
			echo $ret;
			 break;

		case "btn_set_9603_all":
			$reg_9603_val 	= $_GET['reg_9603_val'];
			$ret = ppython("prbs1::btn_set_9603_all", $reg_9603_val);
			echo $ret;
			 break;


		case "btn_get_statistics1":
			$ret = ppython("prbs1::btn_get_statistics1");
			echo $ret;
		  	break;

		case "btn_get_statistics2":
			$ret = ppython("prbs1::btn_get_statistics2");
			echo $ret;
		  	break;

		case "btn_get_uca":
			$ret = ppython("prbs1::btn_get_uca");
			echo $ret;
		  	break;



			default:
			echo "null";
	}

?>